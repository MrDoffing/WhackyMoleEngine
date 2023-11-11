#include "pch.h"
#include "ObjectRoot.h"
#include "ErrorLogger.h"

#include "AnimationObject.h"
#include "MeshObject.h"
#include "MarchingCubeHandler.h"
#include "LightSourceObject.h"
#include "ObjectBranch.h"

DirectX::BoundingBox ObjectRoot::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void ObjectRoot::removeGameObject(size_t idx)
{
	std::shared_ptr<ObjectNode> obj = m_gameObjects->at(idx);
	// unlink from scene
	GameObject* gobj = static_cast<GameObject*>(obj.get());
	gobj->onDestruction();
	obj->setRoot(nullptr);
	//gobj->unlink();
	// remove from class reference list
	int cid = (int)gobj->getClassID();
	if (cid != CLASS_ID_NULL)
	{
		if (m_gameObjects_classIDReference.size() > cid)
		{
			for (int iClassRef = (int)m_gameObjects_classIDReference[cid]->size() - 1; iClassRef >= 0; iClassRef--)
			{
				if (obj == m_gameObjects_classIDReference[cid]->at(iClassRef))
				{
					m_gameObjects_classIDReference[cid]->erase(m_gameObjects_classIDReference[cid]->begin() + iClassRef);
					break;
				}
			}
		}
	}
	else
		ErrorLogger::logWarning("(ObjectRoot::removeGameObject) Failed removing object from class reference list! Has invalid ClassID!");
	// remove from reference lists
	for (size_t iTag = 0; iTag < Taggable::Tag::NrOfTags; iTag++)
	{
		if (gobj->hasTag((Taggable::Tag)iTag))
		{
			for (int iRef = (int)m_gameObjects_tagReference[iTag]->size() - 1; iRef >= 0; iRef--)
			{
				if (obj == m_gameObjects_tagReference[iTag]->at(iRef))
				{
					m_gameObjects_tagReference[iTag]->erase(m_gameObjects_tagReference[iTag]->begin() + iRef);
					break;
				}
			}
		}
	}
	// remove from list
	m_gameObjects->erase(m_gameObjects->begin() + idx);
}

void ObjectRoot::resizeClassIDList(size_t size)
{
	m_gameObjects_classIDReference.resize(size);
	for (size_t i = 0; i < m_gameObjects_classIDReference.size(); i++)
	{
		if (m_gameObjects_classIDReference[i].get() == nullptr)
			m_gameObjects_classIDReference[i] = std::make_shared<std::vector<std::shared_ptr<ObjectNode>>>();
	}
}

void ObjectRoot::registerNode(std::shared_ptr<ObjectNode> node)
{
	if (node.get())
	{
		GameObject* gobj = static_cast<GameObject*>(node.get());
		node->setRoot(this);
		// add to list
		m_gameObjects->push_back(node);
		// add to class id list
		int cid = (int)gobj->getClassID();
		if (cid != CLASS_ID_NULL)
		{
			if (m_gameObjects_classIDReference.size() <= cid)
				resizeClassIDList((size_t)cid + 1);

			m_gameObjects_classIDReference[cid]->push_back(node);
		}
		else
			ErrorLogger::logWarning("(ObjectRoot::addGameObject) Failed adding gameobject to class reference list! ClassID was invalid!");
		// add to reference lists
		for (size_t i = 0; i < Taggable::NrOfTags; i++)
		{
			if (gobj->hasTag((Taggable::Tag)i))
				m_gameObjects_tagReference[i]->push_back(node);
		}

		gobj->onInitilization();
	}
}

void ObjectRoot::unregisterNode(std::shared_ptr<ObjectNode> node)
{
	// find
	for (size_t iObj = 0; iObj < m_gameObjects->size(); iObj++)
	{
		if (node == m_gameObjects->at(iObj))
		{
			removeGameObject(iObj);
		}
	}
}

std::shared_ptr<ObjectNode> ObjectRoot::getGameObject(InstanceID id)
{
	for (size_t i = 0; i < m_gameObjects->size(); i++)
	{
		if (static_cast<GameObject*>(m_gameObjects->at(i).get())->getID() == id)
			return m_gameObjects->at(i);
	}
	return std::shared_ptr<GameObject>();
}

const std::vector<std::shared_ptr<ObjectNode>>* ObjectRoot::getGameObjects()
{
	return m_gameObjects.get();
}

const std::vector<std::shared_ptr<ObjectNode>>* ObjectRoot::getGameObjects(Taggable::Tag tag)
{
	return m_gameObjects_tagReference[tag].get();
}

bool ObjectRoot::load_rootScene(std::string sceneName)
{
	// reset
	ObjectNode::clearChildren();
	// read root scene
	std::ifstream file;
	std::string path = ROOT_SCENE_PATH + sceneName + "." + ROOT_SCENE_ENDIAN;
	file.open(path, std::ios::binary);
	if (file.is_open()) {
		GameObject::read_sceneNode(file);
		file.close();
		m_rootSceneName = sceneName;
		return true;
	}
	ErrorLogger::logWarning("(ObjectRoot::load_rootScene) Failed loading root scene: " + sceneName);
	return false;
}

bool ObjectRoot::save_rootScene(std::string sceneName)
{
	std::ofstream file;
	std::string path = ROOT_SCENE_PATH + sceneName + "." + ROOT_SCENE_ENDIAN;
	file.open(path, std::ios::binary);
	if (file.is_open()) {
		GameObject::write_sceneNode(file);
		file.close();
		return true;
	}
	ErrorLogger::logWarning("(ObjectRoot::save_rootScene) Failed saving root scene: " + sceneName);
	return false;
}

void ObjectRoot::imgui_edit()
{
	ImGui::Text(("Loaded: " + m_rootSceneName).c_str());
	ImGui::InputText("RootScene", &m_editInfo.rootSceneName);
	if (ImGui::Button("Load")) {
		load_rootScene(m_editInfo.rootSceneName);
	}
	ImGui::SameLine();
	if (ImGui::Button("Save")) {
		save_rootScene(m_editInfo.rootSceneName);
	}
}

ObjectRoot::ObjectRoot() : GameObject(Identifier::GetClassID<ObjectRoot>(), PhysicsType::Static)
{
	ObjectNode::setNodeName("Root");
	ObjectNode::m_isRoot = true;
	ObjectNode::setRoot(this);

	m_gameObjects = std::make_shared<std::vector<std::shared_ptr<ObjectNode>>>();
	for (size_t i = 0; i < Taggable::Tag::NrOfTags; i++)
		m_gameObjects_tagReference[i] = std::make_shared<std::vector<std::shared_ptr<ObjectNode>>>();

}
