#pragma once

class Bone
{
public: 

	
private:
	std::string m_name ="";
	int m_id = NULL; //Unique id from fbx 
	int m_index = NULL; // The index used in the shader constant buffer, index saved in vertexBoneData struct in animatedModel;
	std::vector <std::shared_ptr<Bone>> m_children;
	float4x4 m_inverseBindTransform; //Bindtransform in model-space inversed. 

public:
	Bone();
	~Bone();
	//void calculateInverseBindTransform(float4x4 parentBindtransform);

	void setId(int id);
	int getId();

	void setIndex(int index);
	int getIndex();

	void setName(std::string name);
	std::string getName();
	void addChild(std::shared_ptr<Bone> child);
	std::vector<std::shared_ptr<Bone>> getChildren();
	std::shared_ptr<Bone> getChild(int index);
	int getNrOfChildren();

	void setInverseBindTransform(float4x4 transform);
	float4x4 getInverseBindTransform();

};