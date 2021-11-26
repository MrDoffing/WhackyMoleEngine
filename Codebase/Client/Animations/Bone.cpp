#include "pch.h"
#include "Bone.h"

Bone::Bone()
{
	m_inverseBindTransform = float4x4();
}
Bone::~Bone()
{
	for (Bone* child : m_children)
	{
		delete child;
	}
}

void Bone::addChild(Bone* child)
{
	m_children.push_back(child);
}

void Bone::setId(int id)
{
	m_id = id;
}

int Bone::getId()
{
	return m_id;
}

void Bone::setIndex(int index)
{
	m_index = index;
}

int Bone::getIndex()
{
	return m_index;
}

void Bone::setName(std::string name)
{
	m_name = name;
}

std::string Bone::getName()
{
	return m_name;
}

std::vector<Bone*>& Bone::getChildren()
{
	return m_children;
}

Bone* Bone::getChild(int i)
{
	return m_children[i];
}

int Bone::getNrOfChildren()
{
	return (int)m_children.size();
}

void Bone::setInverseBindTransform(float4x4 transform)
{
	m_inverseBindTransform = transform;
}

float4x4 Bone::getInverseBindTransform()
{
	return m_inverseBindTransform;
}


