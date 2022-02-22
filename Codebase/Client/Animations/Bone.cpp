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

Bone* Bone::searchChild(int index, Bone* parent)
{
	if (parent->getIndex() == index)
	{
		std::cout << "Child found: " + parent->getName() << std::endl;
		return parent;
	}

	for (Bone* c : parent->getChildren())
	{
		if (c->getNrOfChildren() > 0)
		{
			Bone * result = searchChild(index, c);
			if (result != nullptr)
				return result;
		}
		else
		{
			if (c->getIndex() == index)
			{
				return c;
			}
		}
	}
	return nullptr;
}

int Bone::getNrOfChildren()
{
	return (int)m_children.size();
}

void Bone::setParent(Bone* parent)
{
	m_parent = parent;
}

Bone* Bone::getParent()
{
	if (m_parent != nullptr)
	{
		return m_parent;
	}
	else
	{
		return nullptr;
	}
}

bool Bone::validParent()
{
	if (m_parent != nullptr)
	{
		return true;
	}
	else
	{
		return false;
	}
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


