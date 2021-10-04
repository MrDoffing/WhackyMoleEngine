#pragma once
#include "SimpleDirectX.h"
#include "fstreamLib.h"

class Transformation 
{
private:
	float3 m_position;
	float3 m_scale;
	float3 m_rotation; // Pitch Yaw Roll
	bool m_propertiesChanged = true;
	float4x4 m_worldMatrix;
	//-- Private Functions --

	void updateMatrix();

	virtual void onTransformChange();

public:
	float3 getPosition() const;
	float3 getScale() const;
	float3 getRotation() const;
	float4x4 getMatrix();
	float4x4 getInversedTransposedMatrix();
	float4x4 getTranslateMatrix() const;
	float4x4 getScalingMatrix() const;
	float4x4 getRotationMatrix() const;	
	float3 getForward() const;  // get transforms's forward direction	
	float3 getUp() const;		// get transforms's up direction	
	float3 getRight() const;    // get transforms's right direction
	virtual void setPosition(float3 position);
	virtual void setScale(float3 scale);
	virtual void setRotation(float3 rotation);
	void setScale(float scale);

	void rescale(float scale);
	void rescale(float3 scale);
	void move(float3 movement);
	/* Multiplication order -> ZXY */
	void rotate(float3 rotation);
	void rotateX(float value);
	void rotateY(float value);
	void rotateZ(float value);
	/* Change rotation to be facing target position. */
	void lookAt(float3 target);
	/* Change rotation to be facing specified direction. */
	void lookTo(float3 direction);

	void stream_write(std::ofstream& file);
	void stream_read(std::ifstream& file);

	void imgui_properties(bool hidePosition = false, bool hideRotation = false, bool hideScale = false);

	Transformation(float3 position = float3(0.), float3 scale = float3(1.), float3 rotation = float3(0.));
	virtual ~Transformation();

};
