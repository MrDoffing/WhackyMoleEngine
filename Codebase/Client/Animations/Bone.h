#pragma once

class Bone
{
private:
	int m_id = NULL;
	std::vector<Bone*> m_children;
	float4x4 m_inverseBindTransform; //Bindtransform in model-space inversed. 

public:
	Bone();
	~Bone();
	//void calculateInverseBindTransform(float4x4 parentBindtransform);

	void setId(int id);
	int getId();

	void addChild(Bone* child);
	std::vector<Bone*> getChildren();
	Bone* getChild(int index);
	int getNrOfChildren();

	void setInverseBindTransform(float4x4 transform);
	float4x4 getInverseBindTransform();

};