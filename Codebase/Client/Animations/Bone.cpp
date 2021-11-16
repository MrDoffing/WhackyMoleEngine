#include "pch.h"
#include "Bone.h"

Bone::Bone(int id, float4x4 localBindTransform)
{
	m_id = id;
	m_localBindTransform = localBindTransform;
}

Bone::Bone()
{

}

Bone::~Bone()
{
}

void Bone::addChild(Bone* child)
{
	m_children.push_back(child);
}

void Bone::calculateInverseBindTransform(float4x4 parentBindTransform)
{
	float4x4 bindTransform = parentBindTransform * m_localBindTransform;
	m_inverseBindTransform = bindTransform.Invert();
	for (Bone* child : m_children) 
	{
		child->calculateInverseBindTransform(bindTransform);
	}
}

void Bone::setId(int id)
{
	m_id = id;
}

void Bone::setBindTransform(float4x4 localBindTransform)
{
	m_localBindTransform = localBindTransform;
}

int Bone::getId()
{
	return m_id;
}


std::vector<Bone*> Bone::getChildren()
{
	return m_children;
}

Bone* Bone::getChild(int i)
{
	return m_children[i];
}

void Bone::setAnimationTransform(float4x4)
{
}

int Bone::getNrOfChildren()
{
	return (int)m_children.size();
}

void Bone::setInverseBindTransform(float4x4 transform)
{
	m_inverseBindTransform = transform;
}

float4x4 Bone::getBindTransform()
{
	return m_localBindTransform;
}
