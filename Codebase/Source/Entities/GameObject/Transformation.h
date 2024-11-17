#pragma once
#include "SimpleDirectX.h"
#include "fstreamLib.h"

class Transformation 
{
private:
	float3 m_position;
	float3 m_scale;
	DirectX::SimpleMath::Quaternion m_rotation;
	bool m_propertiesChanged = true;
	float4x4 m_worldMatrix;
	//-- Private Functions --

	void updateMatrix();

	virtual void onTransformChange();

public:
	float4x4 getMatrix();
	float3 getForward() const;  // get transforms's forward direction	
	float3 getUp() const;		// get transforms's up direction	
	float3 getRight() const;    // get transforms's right direction

	// Translation
	float4x4 getTranslateMatrix() const;
	float3 getPosition() const;
	virtual void setPosition(float3 position);
	void move(float3 movement);

	// Scaling
	float4x4 getScalingMatrix() const;
	float3 getScale() const;
	virtual void setScale(float3 scale);
	void setScale(float scale);
	void rescale(float scale);
	void rescale(float3 scale);

	// Rotation
	float4x4 getRotationMatrix() const;	
	DirectX::SimpleMath::Quaternion getRotation() const;
	virtual void setRotation(DirectX::SimpleMath::Quaternion rotation);
	void setYawPitchRoll(float yaw, float pitch, float roll);
	void rotateByAxis(float3 axis, float angle);
	/* Change rotation to be facing target position. Keeps z rotation at 0, always same resulting rotation. 
		Suitable for character. Rotations that are set repetedly will be consistent*/
	void lookAt(float3 target);
	/* Change rotation to be facing specified direction. */
	void lookTo(float3 direction);
	void turnTopTo(float3 direction);		// turns top to align with direction. No regard for keeping z=0, pretty much random. 
	void turnForwardTo(float3 direction);	// turns front to align with direction.

	void stream_write(std::ofstream& file);
	void stream_read(std::ifstream& file);

	void imgui_properties(bool hidePosition = false, bool hideRotation = false, bool hideScale = false);

	Transformation(float3 position = float3(0.), float3 scale = float3(1.), DirectX::SimpleMath::Quaternion = DirectX::SimpleMath::Quaternion());
	virtual ~Transformation();

};
