#pragma once
#include "GameObject.h"

#define ROOT_SCENE_PATH "Assets/RootScenes/"
#define ROOT_SCENE_ENDIAN "rc"

class ObjectRoot : public GameObject {
private:
	std::string m_rootSceneName;
	std::shared_ptr<std::vector<std::shared_ptr<ObjectNode>>> m_gameObjects;
	std::vector<std::shared_ptr<std::vector<std::shared_ptr<ObjectNode>>>> m_gameObjects_classIDReference;
	std::shared_ptr<std::vector<std::shared_ptr<ObjectNode>>> m_gameObjects_tagReference[Taggable::Tag::NrOfTags];

	struct ImGuiEditInfo {
		std::string rootSceneName;
	} m_editInfo;

private:
	void _draw(const float4x4& matrix) override {}

	void removeGameObject(size_t idx);
	void resizeClassIDList(size_t size);

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	// Only ObjectNode should use this!
	void registerNode(std::shared_ptr<ObjectNode> node);
	// Only ObjectNode should use this!
	void unregisterNode(std::shared_ptr<ObjectNode> node);

	/* Find (linear search) and return gameobject with specified instance id */
	std::shared_ptr<ObjectNode> getGameObject(InstanceID id);
	/* Fetch all gameobjects in the scene */
	const std::vector<std::shared_ptr<ObjectNode>>* getGameObjects();
	/* Fetch gameobjects with a specific tag in the scene */
	const std::vector<std::shared_ptr<ObjectNode>>* getGameObjects(Taggable::Tag tag);
	/* Fetch gameobjects with a specific class in the scene */
	template<typename TYPE>
	const std::vector<std::shared_ptr<TYPE>>* getGameObjects();

	bool load_rootScene(std::string sceneName);
	bool save_rootScene(std::string sceneName);

	void imgui_edit() override;

	ObjectRoot();
};

template<typename TYPE>
inline const std::vector<std::shared_ptr<TYPE>>* ObjectRoot::getGameObjects()
{
	int cid = Identifier::GetClassID<TYPE>();
	if (cid == CLASS_ID_NULL)
	{
		ErrorLogger::logWarning("(ObjectRoot::getGameObjects) Failed fetching gameobject list of specific type! Has Invalid ClassID!");
		return nullptr;
	}
	// resize if to small
	if (cid >= m_gameObjects_classIDReference.size())
		resizeClassIDList((size_t)cid + 1);

	return (std::vector<std::shared_ptr<TYPE>>*)m_gameObjects_classIDReference[cid].get(); // succesful fetch
}