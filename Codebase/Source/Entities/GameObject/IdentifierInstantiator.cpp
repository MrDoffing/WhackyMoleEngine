#include "pch.h"
#include "IdentifierInstantiator.h"

#include "ObjectRoot.h"
#include "MeshObject.h"
#include "AnimationObject.h"
#include "MarchingCubeHandler.h"
#include "LightSourceObject.h"
#include "ObjectBranch.h"
#include "Mineral.h"
#include "ParticleSystem.h"

IdentifierInstantiator IdentifierInstantiator::m_this;

IdentifierInstantiator::IdentifierInstantiator()
{
	// Register order determines class ids. (incrementing order)
	// Identifier objects that are not registered here can still be used but their ClassIDs may wary between applications runs.
	registerClass<MeshObject>();
	registerClass<AnimationObject>();
	registerClass<MarchingCubeHandler>();
	registerClass<LightSourceObject>();
	registerClass<ObjectBranch>();
	registerClass<ObjectRoot>();
	registerClass<Mineral>();
	registerClass<ParticleSystem>();
}

std::shared_ptr<GameObject> IdentifierInstantiator::Create(ClassID cid)
{
	auto it = m_this.m_instantiators.find(cid);
	if (it == m_this.m_instantiators.end())
		return std::shared_ptr<GameObject>();
	else
		return it->second->create();
}
