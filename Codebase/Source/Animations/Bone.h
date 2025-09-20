#pragma once

class Bone
{
private:
	std::string m_name ="";
	int m_id = NULL; //Unique id from fbx 
	int m_index = NULL; // The index used in the shader constant buffer, index saved in vertexBoneData struct in animatedModel;
	std::vector <Bone*> m_children;
	float4x4 m_inverseBindTransform; //Bindtransform in model-space inversed. (Bindtransform: From model origo to bones positon in T-pose) NOTE!!! is RH oriented DX is LH
	Bone* m_parent = nullptr; 
	float4x4 m_currentTransform; //For moving bone with transform

public:
	Bone() = default;
	~Bone();

	void setId(int id);
	int getId();

	void setIndex(int index);
	int getIndex() const;

	void setName(std::string name);
	std::string getName();
	void addChild(Bone* child);
	std::vector<Bone*>& getChildren();
	Bone* getChild(int index);
	Bone* searchChild(int index);
	Bone* searchChild(std::string name);
	int getNrOfChildren() const;

	void setParent(Bone * parent);
	Bone* getParent();
	bool validParent();

	void setInverseBindTransform(float4x4 transform);
	float4x4 getInverseBindTransform();

	void setCurrentTransform(float4x4 transform);
	float4x4 getCurrentTransform();


};