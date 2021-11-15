#pragma once

class Bone
{
private:
	int m_id = NULL;
	std::vector<Bone*> m_children;

	float4x4 m_modelSpaceTransform; //used in vertex shader to transform verticies. Model-space.
	float4x4 m_localBindTransform; //Bone-space transform of the bone, original position in original pose relative to the parent
	float4x4 m_inverseBindTransform; //Bindtransform in model-space inversed. 


public:
	Bone();
	Bone( int id, float4x4 localBindTransform);
	~Bone();

	
	void calculateInverseBindTransform(float4x4 parentBindtransform);

	void setId(int id);
	int getId();
	void setBindTransform(float4x4 localBindTransform);
	float4x4 getBindTransform();

	
	void addChild(Bone* child);
	std::vector<Bone*> getChildren();
	Bone* getChild(int index);
	int getNrOfChildren();

	void setAnimationTransform(float4x4 transform);
	void setInverseBindTransform(float4x4 transform);

};