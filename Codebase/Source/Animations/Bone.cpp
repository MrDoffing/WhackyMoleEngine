#include "pch.h"
#include "Bone.h"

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

int Bone::getIndex() const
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

Bone* Bone::searchChild(int index)
{
	if (getIndex() == index)
	{
		return this;
	}

	for (Bone* c : getChildren())
	{
		Bone* result = c->searchChild(index);
		if (result != nullptr)
			return result;
	}
	return nullptr;
}

Bone* Bone::searchChild(std::string name)
{
	if (getName() == name)
	{
		return this;
	}

	for (Bone* c : getChildren())
	{
		Bone* result = c->searchChild(name);
		if (result != nullptr)
			return result;
	}
	return nullptr;
}

int Bone::getNrOfChildren() const
{
	return (int)m_children.size();
}

void Bone::setParent(Bone* parent)
{
	m_parent = parent;
}

Bone* Bone::getParent()
{
	return m_parent;
}

bool Bone::validParent()
{
	return m_parent != nullptr;
}

void Bone::setInverseBindTransform(float4x4 transform)
{
	m_inverseBindTransform = transform;
}

float4x4 Bone::getInverseBindTransform()
{
	return m_inverseBindTransform;
}

void Bone::setCurrentTransform(float4x4 transform)
{
	m_currentTransform = transform;
}

float4x4 Bone::getCurrentTransform()
{
	return m_currentTransform;
}


